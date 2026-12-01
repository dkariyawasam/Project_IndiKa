EventScript_SetSail::
	closemessage
	delay 20
	fadescreen FADE_TO_BLACK
	special DoSeagallopFerryScene
	waitstate
	end

Seagallop_Text_ChooseDestination::
	.string "Ahoy! Where would you like\n"
	.string "to sail?$"

Seagallop_Text_AllAboard::
	.string "Alright, all aboard!\n"
	.string "We set sail!$"
