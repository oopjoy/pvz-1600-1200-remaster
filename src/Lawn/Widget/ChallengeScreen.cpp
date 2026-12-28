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

#include "GameButton.h"
#include "../../LawnApp.h"
#include "../System/Music.h"
#include "ChallengeScreen.h"
#include "../../Resources.h"
#include "../ToolTipWidget.h"
#include "../System/PlayerInfo.h"
#include "../../PvzpLib/PvzpDebug.h"
#include "../../PvzpLib/PvzpFoley.h"
#include "../../PvzpLib/PvzpCommon.h"
#include "../../PvzpLib/PvzpStringFile.h"
#include "widget/WidgetManager.h"
#include "../../SexyAppFramework/FileSystem.h"
#include "../../SexyAppFramework/imagelib/ImageLib.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <format>
#include <memory>

constinit const ChallengeDefinition gChallengeDefs[NUM_CHALLENGE_MODES] = {
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1, .mChallengeIconIndex = 0, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 0, .mCol = 0, .mChallengeName = "[SURVIVAL_DAY_NORMAL]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_2, .mChallengeIconIndex = 1, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 0, .mCol = 1, .mChallengeName = "[SURVIVAL_NIGHT_NORMAL]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_3, .mChallengeIconIndex = 2, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 0, .mCol = 2, .mChallengeName = "[SURVIVAL_POOL_NORMAL]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_4, .mChallengeIconIndex = 3, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 0, .mCol = 3, .mChallengeName = "[SURVIVAL_FOG_NORMAL]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_5, .mChallengeIconIndex = 4, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 0, .mCol = 4, .mChallengeName = "[SURVIVAL_ROOF_NORMAL]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_1, .mChallengeIconIndex = 5, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 1, .mCol = 0, .mChallengeName = "[SURVIVAL_DAY_HARD]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_2, .mChallengeIconIndex = 6, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 1, .mCol = 1, .mChallengeName = "[SURVIVAL_NIGHT_HARD]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_3, .mChallengeIconIndex = 7, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 1, .mCol = 2, .mChallengeName = "[SURVIVAL_POOL_HARD]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_4, .mChallengeIconIndex = 8, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 1, .mCol = 3, .mChallengeName = "[SURVIVAL_FOG_HARD]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_HARD_STAGE_5, .mChallengeIconIndex = 9, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 1, .mCol = 4, .mChallengeName = "[SURVIVAL_ROOF_HARD]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_1, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 3, .mCol = 0, .mChallengeName = "[SURVIVAL_DAY_ENDLESS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_2, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 3, .mCol = 1, .mChallengeName = "[SURVIVAL_NIGHT_ENDLESS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_3, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_SURVIVAL, .mRow = 2, .mCol = 2, .mChallengeName = "[SURVIVAL_POOL_ENDLESS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_4, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 3, .mCol = 2, .mChallengeName = "[SURVIVAL_FOG_ENDLESS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SURVIVAL_ENDLESS_STAGE_5, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 3, .mCol = 3, .mChallengeName = "[SURVIVAL_ROOF_ENDLESS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS, .mChallengeIconIndex = 0, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 0, .mCol = 0, .mChallengeName = "[WAR_AND_PEAS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING, .mChallengeIconIndex = 6, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 0, .mCol = 1, .mChallengeName = "[WALL_NUT_BOWLING]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_SLOT_MACHINE, .mChallengeIconIndex = 2, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 0, .mCol = 2, .mChallengeName = "[SLOT_MACHINE]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_RAINING_SEEDS, .mChallengeIconIndex = 3, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 0, .mCol = 3, .mChallengeName = "[ITS_RAINING_SEEDS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_BEGHOULED, .mChallengeIconIndex = 1, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 0, .mCol = 4, .mChallengeName = "[BEGHOULED]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL, .mChallengeIconIndex = 8, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 1, .mCol = 0, .mChallengeName = "[INVISIGHOUL]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_SEEING_STARS, .mChallengeIconIndex = 5, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 1, .mCol = 1, .mChallengeName = "[SEEING_STARS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM, .mChallengeIconIndex = 7, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 1, .mCol = 2, .mChallengeName = "[ZOMBIQUARIUM]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_BEGHOULED_TWIST, .mChallengeIconIndex = 20, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 1, .mCol = 3, .mChallengeName = "[BEGHOULED_TWIST]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_LITTLE_TROUBLE, .mChallengeIconIndex = 12, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 1, .mCol = 4, .mChallengeName = "[LITTLE_TROUBLE]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_PORTAL_COMBAT, .mChallengeIconIndex = 15, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 2, .mCol = 0, .mChallengeName = "[PORTAL_COMBAT]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_COLUMN, .mChallengeIconIndex = 4, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 2, .mCol = 1, .mChallengeName = "[COLUMN_AS_YOU_SEE_EM]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA, .mChallengeIconIndex = 17, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 2, .mCol = 2, .mChallengeName = "[BOBSLED_BONANZA]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_SPEED, .mChallengeIconIndex = 18, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 2, .mCol = 3, .mChallengeName = "[ZOMBIES_ON_SPEED]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_WHACK_A_ZOMBIE, .mChallengeIconIndex = 16, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 2, .mCol = 4, .mChallengeName = "[WHACK_A_ZOMBIE]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_LAST_STAND, .mChallengeIconIndex = 21, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 3, .mCol = 0, .mChallengeName = "[LAST_STAND]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_WAR_AND_PEAS_2, .mChallengeIconIndex = 0, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 3, .mCol = 1, .mChallengeName = "[WAR_AND_PEAS_2]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_WALLNUT_BOWLING_2, .mChallengeIconIndex = 6, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 3, .mCol = 2, .mChallengeName = "[WALL_NUT_BOWLING_EXTREME]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_POGO_PARTY, .mChallengeIconIndex = 14, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 3, .mCol = 3, .mChallengeName = "[POGO_PARTY]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_FINAL_BOSS, .mChallengeIconIndex = 19, .mPage = ChallengePage::CHALLENGE_PAGE_CHALLENGE, .mRow = 3, .mCol = 4, .mChallengeName = "[FINAL_BOSS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT, .mChallengeIconIndex = 0, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 3, .mCol = 4, .mChallengeName = "[ART_CHALLENGE_WALL_NUT]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_SUNNY_DAY, .mChallengeIconIndex = 1, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 0, .mCol = 1, .mChallengeName = "[SUNNY_DAY]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_RESODDED, .mChallengeIconIndex = 2, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 0, .mCol = 2, .mChallengeName = "[UNSODDED]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_BIG_TIME, .mChallengeIconIndex = 3, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 0, .mCol = 3, .mChallengeName = "[BIG_TIME]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER, .mChallengeIconIndex = 4, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 0, .mCol = 4, .mChallengeName = "[ART_CHALLENGE_SUNFLOWER]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_AIR_RAID, .mChallengeIconIndex = 5, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 1, .mCol = 0, .mChallengeName = "[AIR_RAID]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_ICE, .mChallengeIconIndex = 6, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 1, .mCol = 1, .mChallengeName = "[ICE_LEVEL]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN, .mChallengeIconIndex = 7, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = -1, .mCol = -1, .mChallengeName = "[ZEN_GARDEN]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY, .mChallengeIconIndex = 8, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 1, .mCol = 3, .mChallengeName = "[HIGH_GRAVITY]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_GRAVE_DANGER, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 1, .mCol = 4, .mChallengeName = "[GRAVE_DANGER]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_SHOVEL, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 2, .mCol = 0, .mChallengeName = "[CAN_YOU_DIG_IT]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_STORMY_NIGHT, .mChallengeIconIndex = 13, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 2, .mCol = 1, .mChallengeName = "[DARK_STORMY_NIGHT]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_BUNGEE_BLITZ, .mChallengeIconIndex = 9, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 2, .mCol = 2, .mChallengeName = "[BUNGEE_BLITZ]" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_SQUIRREL, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 2, .mCol = 3, .mChallengeName = "Squirrel" },
	{ .mChallengeMode = GameMode::GAMEMODE_TREE_OF_WISDOM, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = -1, .mCol = -1, .mChallengeName = "Tree of Wisdom" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_1, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 0, .mCol = 0, .mChallengeName = "[SCARY_POTTER_1]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_2, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 0, .mCol = 1, .mChallengeName = "[SCARY_POTTER_2]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_3, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 0, .mCol = 2, .mChallengeName = "[SCARY_POTTER_3]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_4, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 0, .mCol = 3, .mChallengeName = "[SCARY_POTTER_4]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_5, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 0, .mCol = 4, .mChallengeName = "[SCARY_POTTER_5]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_6, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 1, .mCol = 0, .mChallengeName = "[SCARY_POTTER_6]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_7, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 1, .mCol = 1, .mChallengeName = "[SCARY_POTTER_7]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_8, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 1, .mCol = 2, .mChallengeName = "[SCARY_POTTER_8]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_9, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 1, .mCol = 3, .mChallengeName = "[SCARY_POTTER_9]" },
	{ .mChallengeMode = GameMode::GAMEMODE_SCARY_POTTER_ENDLESS, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 1, .mCol = 4, .mChallengeName = "[SCARY_POTTER_ENDLESS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_1, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 2, .mCol = 0, .mChallengeName = "[I_ZOMBIE_1]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_2, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 2, .mCol = 1, .mChallengeName = "[I_ZOMBIE_2]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_3, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 2, .mCol = 2, .mChallengeName = "[I_ZOMBIE_3]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_4, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 2, .mCol = 3, .mChallengeName = "[I_ZOMBIE_4]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_5, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 2, .mCol = 4, .mChallengeName = "[I_ZOMBIE_5]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_6, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 3, .mCol = 0, .mChallengeName = "[I_ZOMBIE_6]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_7, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 3, .mCol = 1, .mChallengeName = "[I_ZOMBIE_7]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_8, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 3, .mCol = 2, .mChallengeName = "[I_ZOMBIE_8]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_9, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 3, .mCol = 3, .mChallengeName = "[I_ZOMBIE_9]" },
	{ .mChallengeMode = GameMode::GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS, .mChallengeIconIndex = 11, .mPage = ChallengePage::CHALLENGE_PAGE_PUZZLE, .mRow = 3, .mCol = 4, .mChallengeName = "[I_ZOMBIE_ENDLESS]" },
	{ .mChallengeMode = GameMode::GAMEMODE_UPSELL, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = -1, .mCol = -1, .mChallengeName = "Upsell" },
	{ .mChallengeMode = GameMode::GAMEMODE_INTRO, .mChallengeIconIndex = 10, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = -1, .mCol = -1, .mChallengeName = "Intro" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_SCAREDY_DREAM, .mChallengeIconIndex = 22, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 0, .mCol = 0, .mChallengeName = "胆小菇之梦" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_BOWLING_ENDLESS, .mChallengeIconIndex = 23, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 1, .mCol = 2, .mChallengeName = "坚果保龄球极限" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_RANDOM_CONVEYOR, .mChallengeIconIndex = 24, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 2, .mCol = 4, .mChallengeName = "随机传送带" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_ZOMBOTANY_ENDLESS, .mChallengeIconIndex = 25, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 4, .mCol = 0, .mChallengeName = "植物僵尸无尽" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_NIGHT_ROOF, .mChallengeIconIndex = 26, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 4, .mCol = 1, .mChallengeName = "黑夜屋顶" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_COLUMN_ENDLESS, .mChallengeIconIndex = 27, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 4, .mCol = 2, .mChallengeName = "排山倒海极限" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_UNSODDED_SURVIVAL, .mChallengeIconIndex = 28, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 4, .mCol = 3, .mChallengeName = "无草皮无尽" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_LAST_STAND_NIGHT, .mChallengeIconIndex = 29, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 4, .mCol = 4, .mChallengeName = "黑夜坚不可摧" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_LAST_STAND_ROOF, .mChallengeIconIndex = 30, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 5, .mCol = 0, .mChallengeName = "屋顶坚不可摧" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_BOBSLED_EXTREME, .mChallengeIconIndex = 31, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 5, .mCol = 1, .mChallengeName = "冰河雪橇极限" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_AIR_RAID_EXTREME, .mChallengeIconIndex = 32, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 5, .mCol = 2, .mChallengeName = "气球大空袭强化" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_FOREST, .mChallengeIconIndex = 33, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 5, .mCol = 3, .mChallengeName = "DLC: 森林露营" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_SNOWY_FOREST, .mChallengeIconIndex = 34, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 5, .mCol = 4, .mChallengeName = "DLC: 雪夜森林" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_HALLOWEEN, .mChallengeIconIndex = 35, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 6, .mCol = 0, .mChallengeName = "DLC: 万圣节之夜" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_ALLPOOL, .mChallengeIconIndex = 36, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 6, .mCol = 1, .mChallengeName = "DLC: 全泳池大作战" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_HIGHGROUND, .mChallengeIconIndex = 37, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 6, .mCol = 2, .mChallengeName = "DLC: 夜间高台" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_SHOWCASE, .mChallengeIconIndex = 38, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 6, .mCol = 3, .mChallengeName = "DLC: 新植物试炼" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_ENDLESS, .mChallengeIconIndex = 39, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 6, .mCol = 4, .mChallengeName = "DLC: 森林极限试炼" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_HALLOWEEN_HAVOC, .mChallengeIconIndex = 40, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 7, .mCol = 0, .mChallengeName = "DLC: 万圣狂欢夜" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_GIGA_GAUNTLET, .mChallengeIconIndex = 41, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 7, .mCol = 1, .mChallengeName = "DLC: 暗黑橄榄球试炼" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_FROST_FORTRESS, .mChallengeIconIndex = 42, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 7, .mCol = 2, .mChallengeName = "DLC: 冰封堡垒" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_PHANTOM_NIGHT, .mChallengeIconIndex = 43, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 7, .mCol = 3, .mChallengeName = "DLC: 幽灵惊魂夜" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_ALL_STARS, .mChallengeIconIndex = 44, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 7, .mCol = 4, .mChallengeName = "DLC: 全明星大决战" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_COLOSSEUM, .mChallengeIconIndex = 45, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 8, .mCol = 0, .mChallengeName = "DLC: 角斗场试炼" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_STORMY_FOREST, .mChallengeIconIndex = 46, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 8, .mCol = 1, .mChallengeName = "DLC: 暴风雨之森" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_LIGHTNING_STORM, .mChallengeIconIndex = 47, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 8, .mCol = 2, .mChallengeName = "DLC: 雷霆万钧" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_SHRINK_RAY, .mChallengeIconIndex = 48, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 8, .mCol = 3, .mChallengeName = "DLC: 缩小大作战" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_BLOOD_MOON, .mChallengeIconIndex = 49, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 9, .mCol = 0, .mChallengeName = "DLC: 血月万圣夜" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_FROZEN_WOODS, .mChallengeIconIndex = 50, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 9, .mCol = 1, .mChallengeName = "DLC: 极寒森林" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_BEE_SWARM, .mChallengeIconIndex = 51, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 9, .mCol = 2, .mChallengeName = "DLC: 蜂群突击" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_METEOR_NIGHT, .mChallengeIconIndex = 52, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 9, .mCol = 3, .mChallengeName = "DLC: 流星之夜" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_CHECKMATE, .mChallengeIconIndex = 53, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 10, .mCol = 0, .mChallengeName = "DLC: 棋盘对决" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_MIRROR_LAWN, .mChallengeIconIndex = 54, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 10, .mCol = 1, .mChallengeName = "DLC: 镜像草坪" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_VOLT_MORTAR, .mChallengeIconIndex = 55, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 10, .mCol = 2, .mChallengeName = "DLC: 雷炮轰鸣" },
	{ .mChallengeMode = GameMode::GAMEMODE_CHALLENGE_DLC_CHAMPIONS_CUP, .mChallengeIconIndex = 56, .mPage = ChallengePage::CHALLENGE_PAGE_LIMBO, .mRow = 10, .mCol = 3, .mChallengeName = "DLC: 冠军杯总决赛" }
};

ChallengeScreen::ChallengeScreen(LawnApp* theApp, ChallengePage thePage)
{
	mLockShakeX = 0;
	mLockShakeY = 0;
	mPageIndex = thePage;
	mLimboSubPage = 0;
	mApp = theApp;
	if (mPageIndex == CHALLENGE_PAGE_LIMBO && mApp->mGameMode != GameMode::GAMEMODE_ADVENTURE)
	{
		int aModeIdx = static_cast<int>(mApp->mGameMode) - static_cast<int>(GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1);
		if (aModeIdx >= 0 && aModeIdx < NUM_CHALLENGE_MODES)
		{
			const ChallengeDefinition& aLastDef = GetChallengeDefinition(aModeIdx);
			if (aLastDef.mPage == CHALLENGE_PAGE_LIMBO && aLastDef.mRow >= 4)
				mLimboSubPage = aLastDef.mRow / 4;
		}
	}
	mClip = false;
	LoadStandaloneThumbOverrides();
	mCheatEnableChallenges = false;
	mUnlockState = UNLOCK_OFF;
	mUnlockChallengeIndex = -1;
	mUnlockStateCounter = 0;
	mLimboPageUnlocked = false;
	mClickCount = 0;
	mLastClickUpdateCnt = 0;
	mResourceGroups.Acquire("DelayLoad_ChallengeScreen");

	mBackButton = MakeNewButton(ChallengeScreen::ChallengeScreen_Back, this, "[BACK_TO_MENU]", nullptr, Sexy::IMAGE_SEEDCHOOSER_BUTTON2,
		Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW, Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW);
	mBackButton->mTextDownOffsetX = 1;
	mBackButton->mTextDownOffsetY = 1;
	mBackButton->SetLabelColor(Color(42, 42, 90));
	mBackButton->SetLabelHiliteColor(Color(42, 42, 90));
	mBackButton->Resize(18, 568, 111, 26);

	mLimboSubPageButton = MakeNewButton(ChallengeScreen::ChallengeScreen_LimboSubPage, this, "", nullptr, Sexy::IMAGE_SEEDCHOOSER_BUTTON2,
		Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW, Sexy::IMAGE_SEEDCHOOSER_BUTTON2_GLOW);
	mLimboSubPageButton->mTextDownOffsetX = 1;
	mLimboSubPageButton->mTextDownOffsetY = 1;
	mLimboSubPageButton->SetLabelColor(Color(42, 42, 90));
	mLimboSubPageButton->SetLabelHiliteColor(Color(42, 42, 90));
	mLimboSubPageButton->Resize(654, 568, 128, 26);

	for (int aPageIdx = CHALLENGE_PAGE_SURVIVAL; aPageIdx < MAX_CHALLANGE_PAGES; aPageIdx++)
	{
		mPageButton[aPageIdx] = std::make_unique<ButtonWidget>(ChallengeScreen::ChallengeScreen_Page + aPageIdx, this);
		ButtonWidget* aPageButton = mPageButton[aPageIdx].get();
		aPageButton->mDoFinger = true;
		if (aPageIdx == CHALLENGE_PAGE_LIMBO)
			aPageButton->mLabel = mApp->GetString("LIMBO_PAGE_BUTTON", "Limbo Page");
		else
			aPageButton->mLabel = PvzpReplaceNumberString("[PAGE_X]", "{PAGE}", aPageIdx);
		aPageButton->mButtonImage = Sexy::IMAGE_BLANK;
		aPageButton->mOverImage = Sexy::IMAGE_BLANK;
		aPageButton->mDownImage = Sexy::IMAGE_BLANK;
		aPageButton->SetFont(Sexy::FONT_BRIANNETOD12);
		aPageButton->SetLabelColor(Color(255, 240, 0));
		aPageButton->SetLabelHiliteColor(Color(220, 220, 0));
		aPageButton->Resize(200 + 100 * aPageIdx, 540, 100, 75);
	}

	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
	{
		const ChallengeDefinition& aChlDef = GetChallengeDefinition(aChallengeMode);
		mChallengeButtons[aChallengeMode] = std::make_unique<ButtonWidget>(ChallengeScreen::ChallengeScreen_Mode + aChallengeMode, this);
		ButtonWidget* aChallengeButton = mChallengeButtons[aChallengeMode].get();
		aChallengeButton->mDoFinger = true;
		aChallengeButton->mFrameNoDraw = true;
		if (aChlDef.mPage == CHALLENGE_PAGE_CHALLENGE || aChlDef.mPage == CHALLENGE_PAGE_LIMBO || aChlDef.mPage == CHALLENGE_PAGE_PUZZLE)
		{
			const int aVisualRow = (aChlDef.mPage == CHALLENGE_PAGE_LIMBO && aChlDef.mRow >= 0) ? (aChlDef.mRow % 4) : aChlDef.mRow;
			aChallengeButton->Resize(38 + aChlDef.mCol * 155, 93 + aVisualRow * 119, 104, 115);
		}
		else
			aChallengeButton->Resize(38 + aChlDef.mCol * 155, 125 + aChlDef.mRow * 145, 104, 115);
		if (MoreTrophiesNeeded(aChallengeMode))
		{
			aChallengeButton->mDoFinger = false;
			aChallengeButton->mDisabled = true;
		}
	}

	mToolTip = std::make_unique<ToolTipWidget>();
	mToolTip->mCenter = true;
	mToolTip->mVisible = false;
	UpdateButtons();

	if (mApp->mGameMode != GAMEMODE_UPSELL || mApp->mGameScene != SCENE_LEVEL_INTRO)
		mApp->mMusic->MakeSureMusicIsPlaying(MUSIC_TUNE_CHOOSE_YOUR_SEEDS);

	// bool aIsIZombie = false; // Unused
	if (mPageIndex == CHALLENGE_PAGE_SURVIVAL && mApp->mPlayerInfo->mHasNewSurvival)
	{
		SetUnlockChallengeIndex(mPageIndex, false);
		mApp->mPlayerInfo->mHasNewSurvival = false;
	}
	else if (mPageIndex == CHALLENGE_PAGE_CHALLENGE && mApp->mPlayerInfo->mHasNewMiniGame)
	{
		SetUnlockChallengeIndex(mPageIndex, false);
		mApp->mPlayerInfo->mHasNewMiniGame = false;
	}
	else if (mPageIndex == CHALLENGE_PAGE_PUZZLE)
	{
		if (mApp->mPlayerInfo->mHasNewScaryPotter)
		{
			SetUnlockChallengeIndex(mPageIndex, false);
			mApp->mPlayerInfo->mHasNewScaryPotter = false;
		}
		else if (mApp->mPlayerInfo->mHasNewIZombie)
		{
			SetUnlockChallengeIndex(mPageIndex, true);
			mApp->mPlayerInfo->mHasNewIZombie = false;
		}
	}
}

ChallengeScreen::~ChallengeScreen() = default;

void ChallengeScreen::LoadStandaloneThumbOverrides()
{
	std::filesystem::path aBaseDir;
	if (const char* aSdlBase = SDL_GetBasePath())
		aBaseDir = Sexy::PathFromU8(aSdlBase);
	else
		aBaseDir = std::filesystem::current_path();

	auto aLoadDir = [this](const std::filesystem::path& theDir, std::unordered_map<int, std::unique_ptr<Sexy::MemoryImage>>& outMap)
	{
		std::error_code ec;
		if (!std::filesystem::is_directory(theDir, ec))
			return;
		std::vector<std::filesystem::path> aFiles;
		for (const auto& aEntry : std::filesystem::directory_iterator(theDir, ec))
		{
			if (ec) break;
			if (aEntry.is_regular_file(ec))
				aFiles.push_back(aEntry.path());
		}
		std::sort(aFiles.begin(), aFiles.end());

		for (const auto& aPath : aFiles)
		{
			std::string aExt = Sexy::PathToU8(aPath.extension());
			for (char& c : aExt)
				if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
			if (aExt != ".png" && aExt != ".jpg")
				continue;

			std::string aStem = Sexy::PathToU8(aPath.stem());
			size_t aPos = 0;
			while (aPos < aStem.size() && aStem[aPos] >= '0' && aStem[aPos] <= '9')
				++aPos;
			if (aPos == 0 || aPos > 3)
				continue;
			// Must be either all digits ("09") or digits followed by '_' or '-' ("09_bungee_blitz")
			if (aPos < aStem.size() && aStem[aPos] != '_' && aStem[aPos] != '-')
				continue;

			int aIdx = std::stoi(aStem.substr(0, aPos));
			if (aIdx < 0 || aIdx > 128)
				continue;

			std::unique_ptr<ImageLib::Image> aSrc(ImageLib::GetImage(Sexy::PathToU8(aPath), false));
			if (!aSrc || aSrc->GetWidth() <= 0 || aSrc->GetHeight() <= 0 || !aSrc->GetBits())
				continue;

			auto aImg = std::make_unique<Sexy::MemoryImage>(mApp);
			aImg->Create(aSrc->GetWidth(), aSrc->GetHeight());
			std::memcpy(aImg->GetBits(), aSrc->GetBits(),
				static_cast<size_t>(aSrc->GetWidth()) * static_cast<size_t>(aSrc->GetHeight()) * sizeof(uint32_t));
			aImg->mHasAlpha = true;
			aImg->BitsChanged();
			outMap[aIdx] = std::move(aImg);
		}
	};

	aLoadDir(aBaseDir / "hd2x" / "images" / "challenge_thumbs", mChallengeThumbOverrides);
	aLoadDir(aBaseDir / "hd2x_mods" / "expansion" / "thumbs", mChallengeThumbOverrides);
	aLoadDir(aBaseDir / "hd2x_mods" / "dlc" / "thumbs", mChallengeThumbOverrides);
	aLoadDir(aBaseDir / "hd2x" / "images" / "survival_thumbs", mSurvivalThumbOverrides);
}

const ChallengeDefinition& GetChallengeDefinition(int theChallengeMode)
{
	PVZP_ASSERT(theChallengeMode >= 0 && theChallengeMode < NUM_CHALLENGE_MODES);

	[[maybe_unused]] const ChallengeDefinition& aDef = gChallengeDefs[theChallengeMode];  // Unused in Release mode
	PVZP_ASSERT(aDef.mChallengeMode == theChallengeMode + GAMEMODE_SURVIVAL_NORMAL_STAGE_1);

	return gChallengeDefs[theChallengeMode];
}

bool ChallengeScreen::IsScaryPotterLevel(GameMode theGameMode)
{
	return theGameMode >= GAMEMODE_SCARY_POTTER_1 && theGameMode <= GAMEMODE_SCARY_POTTER_ENDLESS;
}

bool ChallengeScreen::IsIZombieLevel(GameMode theGameMode)
{
	return theGameMode >= GAMEMODE_PUZZLE_I_ZOMBIE_1 && theGameMode <= GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS;
}

void ChallengeScreen::SetUnlockChallengeIndex(ChallengePage thePage, bool theIsIZombie)
{
	mUnlockState = UNLOCK_SHAKING;
	mUnlockStateCounter = 100;
	mUnlockChallengeIndex = 0;
	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
	{
		const ChallengeDefinition& aDef = GetChallengeDefinition(aChallengeMode);
		if (aDef.mPage == thePage)
		{
			if (thePage != CHALLENGE_PAGE_PUZZLE || (!theIsIZombie && IsScaryPotterLevel(aDef.mChallengeMode)) || (theIsIZombie && IsIZombieLevel(aDef.mChallengeMode)))
			{
				if (AccomplishmentsNeeded(aChallengeMode) <= 0)
				{
					mUnlockChallengeIndex = aChallengeMode;
				}
			}
		}
	}
}

int ChallengeScreen::MoreTrophiesNeeded(int theChallengeIndex)
{
	const ChallengeDefinition& aDef = GetChallengeDefinition(theChallengeIndex);
	if (mApp->mGameMode == GAMEMODE_UPSELL && mApp->mGameScene == SCENE_LEVEL_INTRO)
	{
		return aDef.mChallengeMode == GAMEMODE_CHALLENGE_FINAL_BOSS ? 1 : 0;
	}

	if (mApp->IsTrialStageLocked())
	{
		if (mPageIndex == CHALLENGE_PAGE_PUZZLE && aDef.mChallengeMode >= GAMEMODE_SCARY_POTTER_4)
		{
			return aDef.mChallengeMode == GAMEMODE_SCARY_POTTER_4 ? 1 : 2;
		}
		else if (mPageIndex == CHALLENGE_PAGE_CHALLENGE && aDef.mChallengeMode >= GAMEMODE_CHALLENGE_RAINING_SEEDS)
		{
			return aDef.mChallengeMode == GAMEMODE_CHALLENGE_RAINING_SEEDS ? 1 : 2;
		}
		else if (mPageIndex == CHALLENGE_PAGE_SURVIVAL && aDef.mChallengeMode >= GAMEMODE_SURVIVAL_NORMAL_STAGE_4)
		{
			return aDef.mChallengeMode == GAMEMODE_SURVIVAL_NORMAL_STAGE_4 ? 1 : 2;
		}
	}

	if (aDef.mPage == CHALLENGE_PAGE_PUZZLE)
	{
		if (IsScaryPotterLevel(aDef.mChallengeMode))
		{
			int aLevelsCompleted = 0;
			for (const ChallengeDefinition& aSPDef : gChallengeDefs)
			{
				if (IsScaryPotterLevel(aSPDef.mChallengeMode) && mApp->HasBeatenChallenge(aSPDef.mChallengeMode))
				{
					aLevelsCompleted++;
				}
			}

			if (aDef.mChallengeMode < GAMEMODE_SCARY_POTTER_4 || mApp->HasFinishedAdventure() || aLevelsCompleted < 3)
			{
				return std::clamp(aDef.mChallengeMode - GAMEMODE_SCARY_POTTER_1 - aLevelsCompleted, 0, 9);
			}
			else
			{
				return aDef.mChallengeMode == GAMEMODE_SCARY_POTTER_4 ? 1 : 2;
			}
		}
		else if (IsIZombieLevel(aDef.mChallengeMode))
		{
			int aLevelsCompleted = 0;
			for (const ChallengeDefinition& aIZDef : gChallengeDefs)
			{
				if (IsIZombieLevel(aIZDef.mChallengeMode) && mApp->HasBeatenChallenge(aIZDef.mChallengeMode))
				{
					aLevelsCompleted++;
				}
			}

			if (aDef.mChallengeMode < GAMEMODE_PUZZLE_I_ZOMBIE_4 || mApp->HasFinishedAdventure() || aLevelsCompleted < 3)
			{
				return std::clamp(aDef.mChallengeMode - GAMEMODE_PUZZLE_I_ZOMBIE_1 - aLevelsCompleted, 0, 9);
			}
			else
			{
				return aDef.mChallengeMode == GAMEMODE_PUZZLE_I_ZOMBIE_4 ? 1 : 2;
			}
		}
	}
	else
	{
		int aIdxInPage = aDef.mRow * 5 + aDef.mCol;
		if ((aDef.mPage == CHALLENGE_PAGE_CHALLENGE || aDef.mPage == CHALLENGE_PAGE_SURVIVAL) && !mApp->HasFinishedAdventure())
		{
			return aIdxInPage < 3 ? 0 : aIdxInPage == 3 ? 1 : 2;
		}
		else
		{
			int aNumTrophies = mApp->GetNumTrophies(aDef.mPage);
			if (aDef.mPage == CHALLENGE_PAGE_LIMBO)
			{
				return 0;
			}
			if (mApp->IsSurvivalEndless(aDef.mChallengeMode))
			{
				return 10 - aNumTrophies;
			}
			if (aDef.mPage == CHALLENGE_PAGE_SURVIVAL || aDef.mPage == CHALLENGE_PAGE_CHALLENGE)
			{
				aNumTrophies += 3;
			}
			else
			{
				PVZP_ASSERT(false);
			}

			return aIdxInPage >= aNumTrophies ? aIdxInPage - aNumTrophies + 1 : 0;
		}
	}

	Sexy::Unreachable();
}

void ChallengeScreen::UpdateButtons()
{
	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
	{
		const ChallengeDefinition& aDef = GetChallengeDefinition(aChallengeMode);
		bool aVisible = (aDef.mPage == mPageIndex && aDef.mRow >= 0 && aDef.mCol >= 0);
		if (aVisible && mPageIndex == CHALLENGE_PAGE_LIMBO)
			aVisible = ((aDef.mRow / 4) == mLimboSubPage);
		mChallengeButtons[aChallengeMode]->SetVisible(aVisible);
	}

	if (mLimboSubPageButton)
	{
		const bool aIsZh = (PvzpStringTranslate("[COST]") != "Cost");
		mLimboSubPageButton->SetVisible(mPageIndex == CHALLENGE_PAGE_LIMBO);
		mLimboSubPageButton->mLabel = (mLimboSubPage == 0)
			? (aIsZh ? "扩展关卡 (2/3)" : "Expansion (2/3)")
			: (mLimboSubPage == 1)
				? (aIsZh ? "DLC 2.0 (3/3)" : "DLC 2.0 (3/3)")
				: (aIsZh ? "经典附加 (1/3)" : "Extra (1/3)");
	}

	const bool aCheatPagingEnabled =
		mApp->mCheatKeys &&
		(mPageIndex == CHALLENGE_PAGE_CHALLENGE ||
		 mPageIndex == CHALLENGE_PAGE_LIMBO);

	for (int aPage = 0; aPage < MAX_CHALLANGE_PAGES; aPage++)
	{
		ButtonWidget* aPageButton = mPageButton[aPage].get();
		const bool aIsCurrentPage = aPage == mPageIndex;

		aPageButton->SetVisible(
			(aPage == CHALLENGE_PAGE_CHALLENGE && aCheatPagingEnabled) ||
			(aPage == CHALLENGE_PAGE_LIMBO &&
			 (aCheatPagingEnabled || mLimboPageUnlocked)));

		aPageButton->SetDisabled(aIsCurrentPage);
		aPageButton->SetLabelColor(
			aIsCurrentPage ? Color(64, 64, 64) : Color(255, 240, 0));
	}
}

int ChallengeScreen::AccomplishmentsNeeded(int theChallengeIndex)
{
	const ChallengeDefinition& aDef = GetChallengeDefinition(theChallengeIndex);
	if (aDef.mPage == ChallengePage::CHALLENGE_PAGE_LIMBO)
		return 0;
	int aTrophiesNeeded = MoreTrophiesNeeded(theChallengeIndex);
	GameMode aGameMode = aDef.mChallengeMode;
	if (mApp->IsSurvivalEndless(aGameMode) && aTrophiesNeeded <= 3 && mApp->GetNumTrophies(CHALLENGE_PAGE_SURVIVAL) < 10 &&
		mApp->HasFinishedAdventure() && !mApp->IsTrialStageLocked()) aTrophiesNeeded = 1;
	return mCheatEnableChallenges ? 0 : aTrophiesNeeded;
}

void ChallengeScreen::DrawButton(Graphics* g, int theChallengeIndex)
{
	ButtonWidget* aChallengeButton = mChallengeButtons[theChallengeIndex].get();
	if (aChallengeButton->mVisible)
	{
		const ChallengeDefinition& aDef = GetChallengeDefinition(theChallengeIndex);
		int aPosX = aChallengeButton->mX;
		int aPosY = aChallengeButton->mY;
		if (aChallengeButton->mIsDown)
		{
			aPosX++;
			aPosY++;
		}

		if (AccomplishmentsNeeded(theChallengeIndex) <= 1)
		{
			// draw the minigame icon on the button
			if (aChallengeButton->mDisabled)
			{
				g->SetColor(Color(92, 92, 92));
				g->SetColorizeImages(true);
			}
			if (theChallengeIndex == mUnlockChallengeIndex)
			{
				if (mUnlockState == UNLOCK_SHAKING)
				{
					g->SetColor(Color(92, 92, 92));
				}
				else if (mUnlockState == UNLOCK_FADING)
				{
					int aColor = PvzpAnimateCurve(50, 25, mUnlockStateCounter, 92, 255, CURVE_LINEAR);
					g->SetColor(Color(aColor, aColor, aColor));
				}
				g->SetColorizeImages(true);
			}

			if (mPageIndex == CHALLENGE_PAGE_SURVIVAL)
			{
				auto it = mSurvivalThumbOverrides.find(aDef.mChallengeIconIndex);
				if (it != mSurvivalThumbOverrides.end() && it->second)
				{
					g->DrawImage(it->second.get(), Rect(aPosX + 13, aPosY + 4, 80, 65), Rect(0, 0, it->second->mWidth, it->second->mHeight));
				}
				else
				{
					g->DrawImageCel(Sexy::IMAGE_SURVIVAL_THUMBNAILS, aPosX + 13, aPosY + 4, aDef.mChallengeIconIndex);
				}
			}
			else
			{
				auto it = mChallengeThumbOverrides.find(aDef.mChallengeIconIndex);
				if (it != mChallengeThumbOverrides.end() && it->second)
				{
					g->DrawImage(it->second.get(), Rect(aPosX + 13, aPosY + 4, 80, 65), Rect(0, 0, it->second->mWidth, it->second->mHeight));
				}
				else
				{
					int aIconIdx = aDef.mChallengeIconIndex;
					if (Sexy::IMAGE_CHALLENGE_THUMBNAILS && aIconIdx >= Sexy::IMAGE_CHALLENGE_THUMBNAILS->mNumCols)
						aIconIdx = 13;
					g->DrawImageCel(Sexy::IMAGE_CHALLENGE_THUMBNAILS, aPosX + 13, aPosY + 4, aIconIdx);
				}
			}

			// draw the button frame
			bool aHighLight = aChallengeButton->mIsOver && theChallengeIndex != mUnlockChallengeIndex;
			g->SetColorizeImages(false);
			g->DrawImage(aHighLight ? Sexy::IMAGE_CHALLENGE_WINDOW : Sexy::IMAGE_CHALLENGE_WINDOW_HIGHLIGHT, aPosX - 6, aPosY - 2);

			// draw the challenge name
			Color aTextColor = aHighLight ? Color(250, 40, 40) : Color(42, 42, 90);
			std::string aName = mApp->GetLocalizedChallengeName(aDef);
			if (aChallengeButton->mDisabled || (theChallengeIndex == mUnlockChallengeIndex && mUnlockState == UNLOCK_SHAKING))
			{
				aName = "?";
			}

			// std::string::size() counts bytes; use the UTF-8 code-point count for the wrap decision.
			int aNameCharLen = 0;
			for (size_t aOffset = 0; ; )
			{
				char32_t aChar = 0;
				if (!UTF8DecodeNext(aName, aOffset, aChar))
					break;
				aNameCharLen++;
			}

			const int aAutoWrapNum = mApp->GetInteger("CHALLENGE_SCREEN_BUTTON_AUTO_WRAP_NUM", 13);
			if (aNameCharLen < aAutoWrapNum)
			{
				PvzpDrawString(g, aName, aPosX + 52, aPosY + 96, Sexy::FONT_BRIANNETOD12, aTextColor, DS_ALIGN_CENTER);
			}
			else
			{
				// Split at a space in the second half, else any space; if none, the whole name stays on one line.
				const int aHalfPosChar = (mPageIndex == CHALLENGE_PAGE_SURVIVAL && !aChallengeButton->mDisabled) ? 7 : (aNameCharLen / 2 - 1);
				size_t aSplitBytePos = std::string::npos;
				size_t aFallbackSpacePos = std::string::npos;
				{
					size_t aOffset = 0;
					char32_t aChar = 0;
					int aCharIdx = 0;
					while (true)
					{
						const size_t aCharStart = aOffset;
						if (!UTF8DecodeNext(aName, aOffset, aChar))
							break;
						if (aChar == U' ')
						{
							if (aCharIdx >= aHalfPosChar)
							{
								aSplitBytePos = aCharStart;
								break;
							}
							if (aFallbackSpacePos == std::string::npos)
								aFallbackSpacePos = aCharStart;
						}
						aCharIdx++;
					}
					if (aSplitBytePos == std::string::npos)
						aSplitBytePos = aFallbackSpacePos;
				}

				size_t aLine1Len;
				size_t aLine2Len;
				if (aSplitBytePos != std::string::npos)
				{
					aLine1Len = aSplitBytePos;
					aLine2Len = aName.size() - aSplitBytePos;
					if (aName[aSplitBytePos] == ' ')
						aLine2Len--;
				}
				else
				{
					aLine1Len = aName.size();
					aLine2Len = 0;
				}

				PvzpDrawString(g, std::string_view(aName).substr(0, aLine1Len), aPosX + 52, aPosY + 88, Sexy::FONT_BRIANNETOD12, aTextColor, DS_ALIGN_CENTER);
				if (aLine2Len > 0)
				{
					const size_t aLine2Offset = (aName[aSplitBytePos] == ' ') ? aSplitBytePos + 1 : aSplitBytePos;
					PvzpDrawString(g, std::string_view(aName).substr(aLine2Offset, aLine2Len), aPosX + 52, aPosY + 102, Sexy::FONT_BRIANNETOD12, aTextColor, DS_ALIGN_CENTER);
				}
			}

			// draw the lock or completion images and the best record text
			uint32_t aRecord = mApp->mPlayerInfo->mChallengeRecords[theChallengeIndex];
			if (theChallengeIndex == mUnlockChallengeIndex)
			{
				Image* aLockImage = Sexy::IMAGE_LOCK;
				if (mUnlockState == UNLOCK_FADING)
				{
					aLockImage = Sexy::IMAGE_LOCK_OPEN;
					g->SetColor(Color(255, 255, 255, PvzpAnimateCurve(25, 0, mUnlockStateCounter, 255, 0, CURVE_LINEAR)));
					g->SetColorizeImages(true);
				}
				PvzpDrawImageScaledF(g, aLockImage, aPosX + 24 + mLockShakeX, aPosY + 9 + mLockShakeY, 0.7f, 0.7f);
				g->SetColorizeImages(false);
			}
			else if (aRecord > 0)
			{
				if (mApp->HasBeatenChallenge(aDef.mChallengeMode))
				{
					g->DrawImage(Sexy::IMAGE_MINIGAME_TROPHY, aPosX - 6, aPosY - 2);
				}
				else if (mApp->IsEndlessScaryPotter(aDef.mChallengeMode) || mApp->IsEndlessIZombie(aDef.mChallengeMode))
				{
					std::string aAchievement = mApp->Pluralize(aRecord, "[ONE_FLAG]", "[COUNT_FLAGS]");
					PvzpDrawString(g, aAchievement, aPosX + 48, aPosY + 48, Sexy::FONT_CONTINUUMBOLD14OUTLINE, Color::White, DS_ALIGN_CENTER);
					PvzpDrawString(g, aAchievement, aPosX + 48, aPosY + 48, Sexy::FONT_CONTINUUMBOLD14, Color(255, 0, 0), DS_ALIGN_CENTER);
				}
				else if (mApp->IsSurvivalEndless(aDef.mChallengeMode))
				{
					std::string aAchievement = PvzpReplaceNumberString("[LONGEST_STREAK]", "{STREAK}", aRecord);
					Rect aRect(aPosX, aPosY + 15, 96, 200);
					PvzpDrawStringWrapped(g, aAchievement, aRect, Sexy::FONT_CONTINUUMBOLD14OUTLINE, Color::White, DS_ALIGN_CENTER);
					PvzpDrawStringWrapped(g, aAchievement, aRect, Sexy::FONT_CONTINUUMBOLD14, Color(255, 0, 0), DS_ALIGN_CENTER);
				}
			}
			else if (aChallengeButton->mDisabled)
			{
				PvzpDrawImageScaledF(g, Sexy::IMAGE_LOCK, aPosX + 24, aPosY + 9, 0.7f, 0.7f);
			}
		}
		else
		{
			g->DrawImage(Sexy::IMAGE_CHALLENGE_BLANK, aPosX, aPosY);
		}
	}
}

void ChallengeScreen::Draw(Graphics* g)
{
	g->SetLinearBlend(true);
	g->DrawImage(Sexy::IMAGE_CHALLENGE_BACKGROUND, 0, 0);

	const bool aIsZh = (PvzpStringTranslate("[COST]") != "Cost");
	std::string aTitleString =
		mPageIndex == CHALLENGE_PAGE_SURVIVAL ? "[PICK_AREA]" :
		mPageIndex == CHALLENGE_PAGE_PUZZLE ? "[SCARY_POTTER]" :
		mPageIndex == CHALLENGE_PAGE_LIMBO
			? (mLimboSubPage == 2
				? (aIsZh ? "DLC 2.0 扩展包" : "DLC 2.0 Pack")
				: (mLimboSubPage == 1
					? (aIsZh ? "扩展关卡包" : "Expansion Pack")
					: (aIsZh ? mApp->GetString("EXTRA_LEVELS_TITLE", "附加关卡") : "Extra Levels")))
			: "[PICK_CHALLENGE]";
	PvzpDrawString(g, aTitleString, 400, 58, Sexy::FONT_HOUSEOFTERROR28, Color(220, 220, 220), DS_ALIGN_CENTER);

	int aTrophiesGot = mApp->GetNumTrophies(mPageIndex);
	int aTrophiesTotal = mPageIndex == CHALLENGE_PAGE_SURVIVAL ? 10 : mPageIndex == CHALLENGE_PAGE_CHALLENGE ? 20 : mPageIndex == CHALLENGE_PAGE_PUZZLE ? 18 : 0;
	if (aTrophiesTotal > 0)
	{
		std::string aTrophyString = std::format("{}/{}", aTrophiesGot, aTrophiesTotal);
		PvzpDrawString(g, aTrophyString, 739, 73, Sexy::FONT_DWARVENTODCRAFT15, Color(255, 240, 0), DS_ALIGN_CENTER);
	}
	PvzpDrawImageScaledF(g, Sexy::IMAGE_TROPHY, 718, 26, 0.5f, 0.5f);

	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
		DrawButton(g, aChallengeMode);

	mToolTip->Draw(g);
}

void ChallengeScreen::Update()
{
	Widget::Update();
	UpdateToolTip();

	if (mUnlockStateCounter > 0) mUnlockStateCounter--;
	if (mUnlockState == UNLOCK_SHAKING)
	{
		if (mUnlockStateCounter == 0)
		{
			mApp->PlayFoley(FOLEY_PAPER);
			mUnlockState = UNLOCK_FADING;
			mUnlockStateCounter = 50;
			mLockShakeX = 0;
			mLockShakeY = 0;
		}
		else
		{
			mLockShakeX = RandRangeFloat(-2, 2);
			mLockShakeY = RandRangeFloat(-2, 2);
		}
	}
	else if (mUnlockState == UNLOCK_FADING && mUnlockStateCounter == 0)
	{
		mUnlockState = UNLOCK_OFF;
		mUnlockStateCounter = 0;
		mUnlockChallengeIndex = -1;
	}

	MarkDirty();
}

void ChallengeScreen::AddedToManager(WidgetManager* theWidgetManager)
{
	Widget::AddedToManager(theWidgetManager);
	AddWidget(mBackButton.get());
	AddWidget(mLimboSubPageButton.get());
	for (const std::unique_ptr<ButtonWidget>& aButton : mPageButton) AddWidget(aButton.get());
	for (const std::unique_ptr<ButtonWidget>& aButton : mChallengeButtons) AddWidget(aButton.get());
}

void ChallengeScreen::RemovedFromManager(WidgetManager* theWidgetManager)
{
	Widget::RemovedFromManager(theWidgetManager);
	RemoveWidget(mBackButton.get());
	RemoveWidget(mLimboSubPageButton.get());
	for (const std::unique_ptr<ButtonWidget>& aButton : mPageButton) RemoveWidget(aButton.get());
	for (const std::unique_ptr<ButtonWidget>& aButton : mChallengeButtons) RemoveWidget(aButton.get());
}

void ChallengeScreen::ButtonPress([[maybe_unused]] int theId)
{
	mApp->PlaySample(Sexy::SOUND_BUTTONCLICK);
}

void ChallengeScreen::ButtonDepress(int theId)
{
	if (theId == ChallengeScreen::ChallengeScreen_Back)
	{
		mApp->KillChallengeScreen();
		mApp->DoBackToMain();
		return;
	}

	if (theId == ChallengeScreen::ChallengeScreen_LimboSubPage)
	{
		mLimboSubPage = (mLimboSubPage + 1) % 3;
		UpdateButtons();
		return;
	}

	int aChallengeMode = theId - ChallengeScreen::ChallengeScreen_Mode;
	if (aChallengeMode >= 0 && aChallengeMode < NUM_CHALLENGE_MODES)
	{
		mApp->KillChallengeScreen();
		mApp->PreNewGame((GameMode)(aChallengeMode + 1), true);
		return;
	}

	int aPageIndex = theId - ChallengeScreen::ChallengeScreen_Page;
	if (aPageIndex >= 0 && aPageIndex < MAX_CHALLANGE_PAGES)
	{
		mPageIndex = (ChallengePage)aPageIndex;
		mLimboSubPage = 0;
		UpdateButtons();
	}
}

void ChallengeScreen::KeyDown(KeyCode theKey)
{
	if (theKey == KeyCode::KEYCODE_ESCAPE)
	{
		ButtonDepress(ChallengeScreen::ChallengeScreen_Back);
	}
}

void ChallengeScreen::UpdateToolTip()
{
	if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive)
	{
		mToolTip->mVisible = false;
		return;
	}

	for (int aChallengeMode = 0; aChallengeMode < NUM_CHALLENGE_MODES; aChallengeMode++)
	{
		const ChallengeDefinition& aDef = GetChallengeDefinition(aChallengeMode);
		ButtonWidget* aChallengeButton = mChallengeButtons[aChallengeMode].get();
		if (aChallengeButton->mVisible && aChallengeButton->mDisabled &&
			aChallengeButton->Contains(mApp->mWidgetManager->mLastMouseX, mApp->mWidgetManager->mLastMouseY) &&
			AccomplishmentsNeeded(aChallengeMode) <= 1)
		{
			mToolTip->mX = aChallengeButton->mWidth / 2 + aChallengeButton->mX;
			mToolTip->mY = aChallengeButton->mY;
			if (MoreTrophiesNeeded(aChallengeMode) > 0)
			{
				std::string aLabel;
				if (mPageIndex == CHALLENGE_PAGE_PUZZLE)
				{
					if (IsScaryPotterLevel(aDef.mChallengeMode))
					{
						if (!mApp->HasFinishedAdventure() && aDef.mChallengeMode == GAMEMODE_SCARY_POTTER_4)
						{
							aLabel = "[FINISH_ADVENTURE_TOOLTIP]";
						}
						else
						{
							aLabel = "[ONE_MORE_SCARY_POTTER_TOOLTIP]";
						}
					}
					else if (IsIZombieLevel(aDef.mChallengeMode))
					{
						if (!mApp->HasFinishedAdventure() && aDef.mChallengeMode == GAMEMODE_PUZZLE_I_ZOMBIE_4)
						{
							aLabel = "[FINISH_ADVENTURE_TOOLTIP]";
						}
						else
						{
							aLabel = "[ONE_MORE_IZOMBIE_TOOLTIP]";
						}
					}
				}
				else if (!mApp->HasFinishedAdventure() || mApp->IsTrialStageLocked())
				{
					aLabel = "[FINISH_ADVENTURE_TOOLTIP]";
				}
				else if (mApp->IsSurvivalEndless(aDef.mChallengeMode))
				{
					aLabel = "[10_SURVIVAL_TOOLTIP]";
				}
				else if (mPageIndex == CHALLENGE_PAGE_SURVIVAL)
				{
					aLabel = "[ONE_MORE_SURVIVAL_TOOLTIP]";
				}
				else if (mPageIndex == CHALLENGE_PAGE_CHALLENGE)
				{
					aLabel = "[ONE_MORE_CHALLENGE_TOOLTIP]";
				}
				else continue;

				mToolTip->SetLabel(aLabel);
				mToolTip->mVisible = true;
				return;
			} // end if (MoreTrophiesNeeded(aChallengeMode) > 0)
		} // end if (label needs to be shown)
	}

	mToolTip->mVisible = false;
}

void ChallengeScreen::MouseDown(int x, int y, int theClickCount)
{
	Widget::MouseDown(x, y, theClickCount);

	if (mLimboPageUnlocked)
		return;

	constexpr uint32_t MAX_GAP_TICKS = 20; // 200 ms at 100 update ticks/sec
	constexpr int CLICKS_NEEDED = 5;

	uint32_t aNow = mApp->mUpdateCount;
	if (aNow - mLastClickUpdateCnt > MAX_GAP_TICKS)
		mClickCount = 0;
	mLastClickUpdateCnt = aNow;
	mClickCount++;
	if (mClickCount >= CLICKS_NEEDED)
	{
		mLimboPageUnlocked = true;
		UpdateButtons();
	}
}
