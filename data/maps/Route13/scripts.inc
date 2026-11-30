Route13_MapScripts::
	map_script MAP_SCRIPT_ON_LOAD, Route13_OnLoad
	map_script MAP_SCRIPT_ON_TRANSITION, Route13_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, Route13_OnFrame
	.byte 0

Route13_OnLoad::
	call Route13_EventScript_UpdateFerry
	end

Route13_OnTransition::
	goto_if_eq VAR_MAP_SCENE_ROUTE13_FERRY, 1, Route13_EventScript_ArrivalReady
	call_if_set FLAG_BIKE_RENTAL_ACTIVE, Route13_EventScript_ForceRentalBike
	end

Route13_EventScript_ForceRentalBike::
	setvar VAR_BIKE_RENTAL_STAGE, 2
	special ForcePlayerOntoBike
	return

Route13_EventScript_RouteSign::
	msgbox Route13_Text_RouteSign, MSGBOX_SIGN
	end

Route13_EventScript_ArrivalReady::
	end

@ Older saves have the new hide flags clear. Only show this dock when all
@ four older docks are hidden, which happens when sailing from Fuchsia.
Route13_EventScript_UpdateFerry::
	setflag FLAG_HIDE_ROUTE13_SEAGALLOP
	setflag FLAG_HIDE_ROUTE13_SAILOR
	goto_if_unset FLAG_HIDE_ROUTE21_NORTH_SEAGALLOP, Route13_EventScript_FerryElsewhere
	goto_if_unset FLAG_HIDE_ROUTE21_SOUTH_SEAGALLOP, Route13_EventScript_FerryElsewhere
	goto_if_unset FLAG_HIDE_ROUTE20_SEAGALLOP, Route13_EventScript_FerryElsewhere
	goto_if_unset FLAG_HIDE_ROUTE19_SEAGALLOP, Route13_EventScript_FerryElsewhere
	clearflag FLAG_HIDE_ROUTE13_SEAGALLOP
	clearflag FLAG_HIDE_ROUTE13_SAILOR
Route13_EventScript_FerryElsewhere::
	return

Route13_OnFrame::
	map_script_2 VAR_MAP_SCENE_ROUTE13_FERRY, 1, Route13_EventScript_PlayerStepOffFerry
	.2byte 0

Route13_EventScript_PlayerStepOffFerry::
	lockall
	applymovement LOCALID_PLAYER, Route13_Movement_PlayerStepOffFerry
	waitmovement 0
	setvar VAR_MAP_SCENE_ROUTE13_FERRY, 0
	releaseall
	end

Route13_Movement_PlayerStepOffFerry::
	walk_up
	step_end

Route13_EventScript_SeagallopSailor::
	lock
	faceplayer
	textcolor NPC_TEXT_COLOR_NEUTRAL
	msgbox Route13_Text_SeagallopSailorGreeting, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, Route13_EventScript_SailToFuchsia
	release
	end

Route13_EventScript_SailToFuchsia::
	msgbox Route19_Text_SeagallopSailorAllAboard
	setflag FLAG_HIDE_ROUTE13_SEAGALLOP
	setflag FLAG_HIDE_ROUTE13_SAILOR
	clearflag FLAG_HIDE_ROUTE19_SEAGALLOP
	clearflag FLAG_HIDE_ROUTE19_SAILOR
	setvar VAR_MAP_SCENE_ROUTE19, 1
	setvar VAR_0x8004, SEAGALLOP_ROUTE13
	setvar VAR_0x8006, SEAGALLOP_ROUTE19_FUCHSIA_SHORE
	goto EventScript_SetSail
	end

Route13_EventScript_WestSign::
	msgbox Route13_Text_WestSign, MSGBOX_SIGN
	end
