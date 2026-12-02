MtMoon_B1F_MapScripts::
	.byte 0

.include "data/maps/MtMoon_B1F/text.inc"


MtMoon_B1F_EventScript_Brock::
	lock
	faceplayer
	goto_if_ge VAR_BROCK_TRIAL_STATE, 3, MtMoon_BrockGone
	goto_if_lt VAR_BROCK_TRIAL_STATE, 2, MtMoon_BrockFirstMeeting
	goto MtMoon_BrockWaitingForShard

MtMoon_BrockFirstMeeting::
	logbookmenu LOGBOOK_MENU_UNLOCK_QUEST, QUEST_GYM_LEADER_TRIALS
	logbookmenu LOGBOOK_MENU_SET_ACTIVE, QUEST_GYM_LEADER_TRIALS
	sublogbookmenu LOGBOOK_MENU_UNLOCK_QUEST, QUEST_GYM_LEADER_TRIALS, SUB_QUEST_BROCK
	setvar VAR_BROCK_TRIAL_STATE, 2
	msgbox MtMoon_Text_BrockFirstMeeting
	release
	end

MtMoon_BrockWaitingForShard::
	checkitem ITEM_HELIX_FOSSIL_SHARD, 1
	goto_if_eq VAR_RESULT, TRUE, MtMoon_BrockSawHelixShard
	checkitem ITEM_DOME_FOSSIL_SHARD, 1
	goto_if_eq VAR_RESULT, TRUE, MtMoon_BrockSawDomeShard
	msgbox MtMoon_Text_BrockStillSearching
	release
	end

MtMoon_BrockSawHelixShard::
	applymovement LOCALID_MTMOON_BROCK, Common_Movement_ExclamationMark
	waitmovement 0
	waitfieldeffect FLDEFF_EXCLAMATION_MARK_ICON
	delay 12
	msgbox MtMoon_Text_BrockSawHelixShard
	giveitem_msg MtMoon_Text_BrockGaveDartShard, ITEM_DART_FOSSIL_SHARD, 1
	msgbox MtMoon_Text_BrockReturnToGym
	closemessage
	setvar VAR_BROCK_TRIAL_STATE, 3
	goto_if_eq VAR_FACING, DIR_NORTH, MtMoon_BrockLeavesNorth
	goto_if_eq VAR_FACING, DIR_SOUTH, MtMoon_BrockLeavesWestSouthEast
	goto_if_eq VAR_FACING, DIR_WEST, MtMoon_BrockLeavesNorth
	goto_if_eq VAR_FACING, DIR_EAST, MtMoon_BrockLeavesNorth
	end

MtMoon_BrockSawDomeShard::
	applymovement LOCALID_MTMOON_BROCK, Common_Movement_ExclamationMark
	waitmovement 0
	waitfieldeffect FLDEFF_EXCLAMATION_MARK_ICON
	delay 12
	msgbox MtMoon_Text_BrockSawDomeShard
	giveitem_msg MtMoon_Text_BrockGaveHasteShard, ITEM_HASTE_FOSSIL_SHARD, 1
	msgbox MtMoon_Text_BrockReturnToGym
	closemessage
	setvar VAR_BROCK_TRIAL_STATE, 3
	goto_if_eq VAR_FACING, DIR_NORTH, MtMoon_BrockLeavesNorth
	goto_if_eq VAR_FACING, DIR_SOUTH, MtMoon_BrockLeavesWestSouthEast
	goto_if_eq VAR_FACING, DIR_WEST, MtMoon_BrockLeavesNorth
	goto_if_eq VAR_FACING, DIR_EAST, MtMoon_BrockLeavesNorth
	end

MtMoon_BrockLeavesNorth::
	applymovement LOCALID_MTMOON_BROCK, MtMoon_Movement_BrockLeaveNorth
	waitmovement 0
	goto MtMoon_BrockFinishLeave

MtMoon_BrockLeavesWestSouthEast::
	applymovement LOCALID_MTMOON_BROCK, MtMoon_Movement_BrockLeaveWestSouthEast
	waitmovement 0
	goto MtMoon_BrockFinishLeave

MtMoon_BrockFinishLeave::
	setvar VAR_BROCK_TRIAL_STATE, 3
	clearflag FLAG_HIDE_PEWTER_CITY_GYM_BROCK
	setflag FLAG_HIDE_MT_MOON_BROCK
	removeobject LOCALID_MTMOON_BROCK
	return

MtMoon_Movement_BrockLeaveNorth::
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

MtMoon_Movement_BrockLeaveWestSouthEast::
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

MtMoon_BrockGone::
	release
	end
